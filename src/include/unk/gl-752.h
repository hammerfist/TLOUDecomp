// gamelib TU 752. NOT an original header. Owner pending8. Layouts inferred from accesses.
#pragma once
#include <stdio.h>
#include <string.h>
#include <time.h>
#include "unk/job.h"
#include "unk/nd-frame-state.h"

int64_t GetCurrentFrameNumber();
int sub_0a4ea40(const char*);
U32 sub_0754e60(U32, U32);
U32 StringToStringId(const char*, bool);
U32 sub_0df7a60(const void*);
void sub_0b30900(Unk_GfxContext*, void*, U32, I32);
void sub_0b309c0(Unk_GfxContext*, void*, U32, U32);
void sub_0b2fd60(Unk_GfxContext*);
void sub_0b90ea0(void*, Unk_GfxContext*, U32, U8, U8, float, float, float, float);
void MergeToHiresBuffer(Unk_GfxContext*, const Unk_RenderCamera*, void*, bool);
Unk_JobHandle* sub_0c6a5e0(const char*, U32, const char*, I64);
void sub_0c6a740(Unk_JobHandle*);

extern U8 g_1a79368[];

extern Unk_CutsceneCapture g_163a6e0;
extern Unk_CaptureSaveJob g_163a760;
extern Unk_CaptureSavePng g_163ab88;
extern Unk_JobNameRecord g_163abc0, g_163abd8;

struct CaptureFrame {
    I64 frame;
    U32 cutscene;
    U64 width, height;
    const U8* pass;
    char* path;
};
struct CaptureWork {
    Unk_CaptureSaveJob* job;
    Unk_JobHandle* ready;
    U8* target;
    char* path;
};

inline void* operator new(size_t, void* p) noexcept { return p; }
