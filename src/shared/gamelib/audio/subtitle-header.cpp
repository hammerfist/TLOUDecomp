// subtitle-header.cpp
//
// TU 720 (0x6fb7a0..0x6fb9d2, 2 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/subtitle-header.cpp
//
// GetSubtitleInfo [N] finds the sound stream of a sound-effect process ('pSfxProc' [N],
// sfx-process.cpp) given by handle, and copies the 0x20-byte subtitle header ('SUBT',
// version 1) from the start of the stream data, plus optionally one 16-byte line entry.
// The stream key comes from the process snapshot when it is valid, otherwise from the
// process itself.  Returns whether the header has lines.  Type names are placeholders.
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "unk/process.h"     // Process, ProcessSnapshot, Unk_ProcessFromHandle, Unk_TypeRecordIsA
#include "unk/ndlib-io.h"    // Unk_SndStreamContext, sub_0a42d70 / sub_0a42da0 / sub_0a42e90
#include "unk/assert.h"      // RECON_ASSERT
#include "unk/sfx-process.h"  // Unk_SfxProcess, Unk_GetSfxSnapshot

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/subtitle-header.cpp";

// Header at the start of the stream data (0x20 bytes), followed by 16-byte line entries.
struct Unk_SubtitleHeader
{
    U32 m_magic;      // +0x00 [V] 'SUBT'
    U32 field_04;
    U8  m_version;    // +0x08 [V] 1
    U8  pad_09[3];
    U32 field_0c;     // +0x0c [V] must be non-zero
    U32 field_10;
    U32 field_14;     // +0x14 [V]
    U32 field_18;
    U32 m_numLines;   // +0x1c [V]
};
struct Unk_SubtitleLine
{
    U32 m_data[4];
};

static const U32 kSubtitleMagic = 0x54425553;   // 'SUBT'

bool GetSubtitleInfo(Unk_ProcessHandleRec* pRec, U32 id, Unk_SubtitleHeader* pOut,
                     I32 lineIndex, Unk_SubtitleLine* pOutLine);

// @func 0x006fb7a0
bool sub_06fb7a0(Unk_ProcessHandleRec* pRec, U32 id, Unk_SubtitleHeader* pOut)
{
    return GetSubtitleInfo(pRec, id, pOut, -1, NULL);
}

// @func 0x006fb7b0
bool GetSubtitleInfo(Unk_ProcessHandleRec* pRec, U32 id, Unk_SubtitleHeader* pOut,
                     I32 lineIndex, Unk_SubtitleLine* pOutLine)
{
    memset(pOut, 0, sizeof(*pOut));
    if (pRec && id) {
        Process* pProc = pRec->m_pProcess;
        if (pProc && pProc->field_8c == id && Unk_TypeRecordIsA(pProc->field_38, g_1622050)) {
            U32 key;
            const ProcessSnapshot* pSnapshot = Unk_GetSfxSnapshot(pProc);
            if (pSnapshot) {
                key = Unk_SfxSnapshotKey(pSnapshot);
            } else {
                Unk_SfxProcess* pSfxProc = sub_06fff20(Unk_ProcessFromHandle(pRec, id));
                RECON_ASSERT(pSfxProc, "pSfxProc", s_file, "GetSubtitleInfo", 0x44);
                key = sub_0701950(pSfxProc);
                pSfxProc->vf_190();
            }
            if (key) {
                sub_0a42d70();
                Unk_SndStreamContext* pCtx = sub_0a42e90(key);
                if (pCtx && pCtx->field_18 && (U32)pCtx->field_20 >= sizeof(Unk_SubtitleHeader)) {
                    const Unk_SubtitleHeader* pHdr = (const Unk_SubtitleHeader*)pCtx->field_18;
                    if (pHdr->m_magic == kSubtitleMagic && pHdr->m_version == 1 && pHdr->field_0c) {
                        *pOut = *pHdr;
                        if (pOutLine) {
                            if (lineIndex >= 0 && (U32)lineIndex < pHdr->m_numLines)
                                *pOutLine = ((const Unk_SubtitleLine*)(pHdr + 1))[lineIndex];
                            else
                                *pOutLine = Unk_SubtitleLine();
                        }
                    }
                }
                sub_0a42da0();
            }
        }
    }
    return pOut->field_14 != 0 || pOut->m_numLines != 0;
}
