// Network player profile storage and thread state. INFERRED types from
// 0x3a5b40, 0x3a5e30 and 0x3a7ff0. The buffers cover the full signed record.
#pragma once
#include "unk/game-net.h"
#include "unk/sce-net.h"
#include "unk/ndlib-io.h"
#include "unk/corelib-memory.h"
#include "unk/assert.h"
#include "unk/msg.h"
#include "unk/text.h"
#include "../../shared/corelib/system/platform/thread-ps4.h"
#include <stdio.h>
#include <string.h>
#include <stddef.h>

struct Unk_ProfileBlock {
    U32 version;
    U32 length;
    U8 bytes[0x5020];
};
struct Unk_NetPlayerData {
    U8 pad[0xc8];
    Unk_ProfileBlock active, remote, lan;
    I32 publishState;
    I32 connectState;
    U8 pad2[8];
    Unk_Thread thread;
    volatile U32 pending;
    U8 isSlave;
};
static_assert(sizeof(Unk_ProfileBlock)==0x5028,"profile size");
static_assert(offsetof(Unk_NetPlayerData,thread)==0xf150,"thread offset");
static_assert(sizeof(Unk_NetPlayerData)==0xf170,"player stride");
extern Unk_NetPlayerData g_15a3ca0[2];
extern U32 g_15a3b80[8];
extern char g_15a3ba0[256];
extern U32 g_159bb60;
extern char g_159bb70[0x8000];
extern const char g_1512a58[];
U64 NetCryptAndSign(U8*,U64);
I32 NetDecryptAndVerify(U8*,U64);
const void* sub_0bc4d50(U32,U32,const void*);
int sub_0990510(const char*,const char*,char*,int);
int sub_09900f0(const char*,const char*,const char*,int);
I32 sub_098a040(const char*,I32,void*,I32);
I32 sub_098a2f0(const void*,I32,char*,I32,void*);
void FreeThreadAllocStack();
void* sub_03a61d0(void*);
void* sub_03a61e0(void*);
void* sub_03a6d90(void*);
void* sub_03a6dc0(void*);
I32 sub_03a63e0(Unk_NetPlayerData*);
bool sub_03a6850(Unk_NetPlayerData*);
bool sub_03a6e60(Unk_NetPlayerData*);
bool sub_03a69a0(Unk_NetPlayerData*,char*,I32);
