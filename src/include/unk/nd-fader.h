#pragma once
#include "unk/process.h"
#include "unk/process-handle.h"
#include "unk/startup.h"
#include "unk/ndlib-util.h"
#include "unk/ndlib-io.h"
#include "unk/ndlib-water.h"
#include "unk/bound-frame.h"
struct Unk_RenderOptions;
extern U8 g_181a770[],g_1a85e50[];
extern float g_1a7f6f8[2],g_1a7f700[2],g_1520540,g_1526220;
extern Unk_ProcessHandle g_1a7f708;
extern Unk_TypeRecord g_1a7f718;
void sub_0c1a240(void*,I32,const Locator*);
bool sub_0aebb60(const Unk_RenderOptions*);
void sub_0bcbaa0(float*,const float*);
void sub_0bca190(float*,const float*,U32,void*,float);
