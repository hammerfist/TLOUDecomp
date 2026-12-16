// Reconstruction of TU 328 (0x2839b0..0x283a68, 1 function) by opus-night.
// No source-path string; the TU follows t1ps4/game/anim/plugins/leg-ik-solver.plugin.cpp (TU 327),
// whose solver entry sub_0283790 it calls, so it is a game anim TU of unknown name.
#include <stddef.h>
#include <stdint.h>

#include "unk/game-anim.h"   // Unk_LegIkPluginData, Unk_LegIkJobArgs, Unk_PluginStatus, sub_0283790

// File-local views of the 0xa0 output bytes, as the image copies them: four unaligned 16-byte rows,
// a 0x50-byte block copied as one aggregate, and a last 16-byte row [V 0x2839e4..0x283a4d].  Their
// types are INFERRED.
struct Unk_LegIkOutRow   { float m_v[4]; };
struct Unk_LegIkOutBlock { U8 m_bytes[0x50]; };
struct Unk_LegIkOut
{
    Unk_LegIkOutRow   m_row[4];   // +0x00
    Unk_LegIkOutBlock m_block;    // +0x40
    Unk_LegIkOutRow   m_last;     // +0x90
};

// @func 0x002839b0
// Leg-IK plugin job: solve, clear the output word +0x3c0, copy the 0xa0 output bytes to pOut, and
// report status 0.
Unk_PluginStatus sub_02839b0(void* a, void* b, void* c, const Unk_LegIkJobArgs* pArgs)
{
    U8* pOut = pArgs->m_pOut;
    Unk_LegIkPluginData* pData = pArgs->m_pData;
    // Q14: pXform read into a local before the call; the image loads +0x10 before +0x08.
    const Unk_Mat44* pXform = pArgs->m_pXform;
    sub_0283790(pArgs->m_pChain, pXform, pData, pOut);
    *(uint32_t*)(pData->m_out + 0x50) = 0;   // +0x3c0
    Unk_LegIkOut* pDst = (Unk_LegIkOut*)pOut;
    const Unk_LegIkOut* pSrc = (const Unk_LegIkOut*)pData->m_out;
    pDst->m_row[0] = pSrc->m_row[0];
    pDst->m_row[1] = pSrc->m_row[1];
    pDst->m_row[2] = pSrc->m_row[2];
    pDst->m_row[3] = pSrc->m_row[3];
    pDst->m_block = pSrc->m_block;
    pDst->m_last = pSrc->m_last;
    Unk_PluginStatus status;
    status.m_code = 0;
    return status;
}
