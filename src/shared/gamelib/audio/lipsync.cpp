// lipsync.cpp
//
// TU 722 (0x6fc4f0..0x6fc7fb, 2 functions).  Reconstruction by claude-opus.
// Original path (assert file string):
//   c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/lipsync.cpp
//
// GetLipsyncArticulation [N] returns the lip-sync frame of a playing sound-effect process
// (given by handle) at its current stream time.  The frames are a big-endian table in the
// stream's second buffer: header 'LIPS' (version 1, frame count at +0xc), then 16-byte
// frames whose first word is the start time in milliseconds; sub_06fc680 binary-searches
// it.  Type names are placeholders.
#include <stddef.h>
#include <stdint.h>

#include "unk/process.h"       // Process, Unk_ProcessFromHandle, Unk_TypeRecordIsA
#include "unk/ndlib-io.h"      // Unk_SndStreamContext, sub_0a42d70 / sub_0a42da0 / sub_0a42e90
#include "unk/assert.h"        // RECON_ASSERT
#include "unk/sfx-process.h"   // Unk_SfxProcess, Unk_GetSfxSnapshot

static const char s_file[] =
    "c:/perforce/discbot02/t1ps4final-1.11/shared/src/gamelib/audio/lipsync.cpp";

static const U32 kLipsyncMagic = 0x5350494c;   // 'LIPS'

// One frame, as returned (time converted to native order, the rest raw).
struct Unk_LipsyncFrame
{
    U32 m_timeMs;     // +0x00 big-endian in the table
    U8  m_data[12];   // +0x04 articulation (UNRESOLVED layout)
};
struct Unk_LipsyncHeader
{
    U32 m_magic;       // +0x00 [V] 'LIPS'
    U32 field_04;
    U8  m_version;     // +0x08 [V] 1
    U8  pad_09[3];
    U32 m_numFrames;   // +0x0c [V] big-endian, non-zero
};

static inline U32 Unk_LoadBE32(const void* p)
{
    return __builtin_bswap32(*(const U32*)p);
}

// @func 0x006fc680
// INFERRED: frame of stream `key` at `time` seconds; {-1, 0} when none.
Unk_LipsyncFrame sub_06fc680(U32 key, float time)
{
    Unk_LipsyncFrame result;
    result.m_timeMs = 0xffffffff;
    *(U32*)&result.m_data[0] = 0;
    *(U64*)&result.m_data[4] = 0;
    if (key == 0 || !(time >= 0.0f))
        return result;

    sub_0a42d70();
    Unk_SndStreamContext* pCtx = sub_0a42e90(key);
    if (pCtx && pCtx->field_08 && (U32)pCtx->field_10 >= sizeof(Unk_LipsyncHeader)) {
        const Unk_LipsyncHeader* pHdr = (const Unk_LipsyncHeader*)pCtx->field_08;
        if (pHdr->m_magic == kLipsyncMagic && pHdr->m_numFrames && pHdr->m_version == 1) {
            const Unk_LipsyncFrame* pFrames = (const Unk_LipsyncFrame*)(pHdr + 1);
            const U32 timeMs = (U32)(I64)(time * 1000.0f);
            I32 lo = 0;
            I32 hi = (I32)__builtin_bswap32(pHdr->m_numFrames) - 1;
            I32 found = lo;
            while (lo <= hi) {
                const I32 mid = (lo + hi) / 2;
                const U32 next = mid < hi ? Unk_LoadBE32(&pFrames[mid + 1].m_timeMs) : 0xffffffff;
                if (timeMs >= next) {
                    lo = mid + 1;
                    found = lo;
                    continue;
                }
                if (timeMs >= Unk_LoadBE32(&pFrames[mid].m_timeMs)) {
                    found = mid;
                    break;
                }
                hi = mid - 1;
                found = lo;
            }
            if (found <= hi) {
                result = pFrames[found];
                result.m_timeMs = __builtin_bswap32(result.m_timeMs);
            }
        }
    }
    sub_0a42da0();
    return result;
}

// @func 0x006fc4f0
Unk_LipsyncFrame GetLipsyncArticulation(Unk_ProcessHandleRec* pRec, U32 id)
{
    U32 key = 0;
    float time = -1.0f;
    if (pRec && id) {
        Process* pProc = pRec->m_pProcess;
        if (pProc && pProc->field_8c == id && Unk_TypeRecordIsA(pProc->field_38, g_1622050)) {
            if (const ProcessSnapshot* pSnapshot = Unk_GetSfxSnapshot(pProc)) {
                key = Unk_SfxSnapshotKey(pSnapshot);
                time = Unk_SfxSnapshotTime(pSnapshot);
            } else {
                Unk_SfxProcess* pProcess = sub_06fff20(Unk_ProcessFromHandle(pRec, id));
                RECON_ASSERT(pProcess, "pProcess", s_file, "GetLipsyncArticulation", 0x70);
                key = sub_0701950(pProcess);
                time = sub_0701930(pProcess);
            }
        }
    }
    return sub_06fc680(key, time);
}
