// TU394, additional net.cpp functions. See also game-net.h.
#pragma once
#include "unk/net-clip-pages.h"
#include "unk/game-player.h"
#include "unk/game-ai.h"
#include "unk/corelib-memory.h"
#include "unk/ndlib-io.h"
#include "unk/sce-kernel-io.h"
#include <stdio.h>
#include <string.h>
#include <math.h>

int sub_09912f0(const char*,int64_t*);
extern "C" int sceKernelRename(const char*,const char*);
Locator sub_074a020(I32);
bool sub_03919c0(void*,BoundFrame*,float*);
void sub_03380e0();
void sub_0402be0(void*);
