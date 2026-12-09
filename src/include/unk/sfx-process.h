// sfx-process.h
//
// Declarations from gamelib/audio/sfx-process.cpp (TU 724) used by other audio TUs
// (subtitle-header.cpp, lipsync.cpp).  NOT an original header.  The sound-effect
// process class name is not in the image ('pSfxProc' is assert text); placeholders.
#ifndef UNK_SFX_PROCESS_H
#define UNK_SFX_PROCESS_H

#include "unk/process.h"   // Process, ProcessSnapshot, Unk_TypeRecordIsA

class Unk_SfxProcess : public Process
{
public:
    virtual void vf_180();
    virtual void vf_188();
    virtual void vf_190();   // +0x190 called by subtitle-header.cpp after reading the stream key
};

extern uint8_t  g_1622050[];                        // type record of the sound-effect process
void*           sub_0700020();                      // 0x700020 type record of its snapshot (&g_16220f0)
Unk_SfxProcess* sub_06fff20(Process* pProcess);     // 0x6fff20 checked downcast
float           sub_0701930(Unk_SfxProcess* p);     // 0x701930 stream time (+0x150 looked up in g_1622210) [I]
U32             sub_0701950(Unk_SfxProcess* p);     // 0x701950 stream key  (+0x150 looked up in g_1622210)

// Snapshot of a sound-effect process (Process +0x80) when it is valid and of the sound
// snapshot type, else NULL.  Inlined in the image (subtitle-header.cpp, lipsync.cpp):
// +0x80 is read again after sub_0a73a90 and the type bit is tested with a shifted mask.
// The derived snapshot keeps the stream key at +0x54 and the time at +0x58.  INFERRED helper.
static inline const ProcessSnapshot* Unk_GetSfxSnapshot(const Process* pProc)
{
    if (pProc->field_80 && sub_0a73a90((const ProcessSnapshot*)pProc->field_80)) {
        const U64 index = *(const U32*)((const U8*)sub_0700020() + 0x14);
        const ProcessSnapshot* p = (const ProcessSnapshot*)pProc->field_80;
        if (p && (((const U64*)((const U8*)p->m_pTypeRecord + 0x20))[index >> 6] &
                  (1ull << (index & 63))))
            return p;
    }
    return NULL;
}
static inline U32 Unk_SfxSnapshotKey(const ProcessSnapshot* p)
{
    return *(const U32*)((const U8*)p + 0x54);
}
static inline float Unk_SfxSnapshotTime(const ProcessSnapshot* p)
{
    return *(const float*)((const U8*)p + 0x58);
}

// audiospline.cpp (TU 727), declared for catmull-rom-manager.cpp (o55-gspl-1).  Roles INFERRED:
// the audio-spline registry g_162a420 adds a spline with its bounding sphere / removes it.
struct Unk_CatmullRom;
struct Unk_Vec4;
extern U8 g_162a420[];
void sub_072bfa0(void* pRegistry, Unk_CatmullRom* pSpline, const Unk_Vec4* pSphere);
void sub_072c3d0(void* pRegistry, Unk_CatmullRom* pSpline);

// sfx-process.cpp (TU 724), declared by o55-greg-1 for region.cpp (0x805390): build the spawn
// info of a sound process for a region in place (caller storage, at most 0x228 bytes) [V];
// roles [I].  0x704540 never reads rsi.
struct Unk_Region;
void sub_0704380(void* pInfo, uint32_t id, Unk_Region* pRegion, uint32_t flags);
void sub_0704540(void* pInfo, uint32_t id, int32_t voxLine, Unk_Region* pRegion, uint32_t flags);

#endif // UNK_SFX_PROCESS_H
