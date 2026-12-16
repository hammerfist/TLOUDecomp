#pragma once
#include "unk/sce-net.h"
#include "unk/corelib-memory.h"
struct Unk_Block1047 { void* data; size_t size; };
struct Unk_Params1047 { uint32_t mode; uint32_t pad_04; uint64_t pad[4]; };   // mode is a dword store [V 0x9ac1e3]
extern Unk_Block1047 g_16fa8f8,g_16fa908;
int sub_0cdff70(unsigned,Unk_Block1047*);
int sub_0ce4b70(int,int,void*);
int sub_0ce4a00(int,const void*);
int sub_0ce1720(int,int,const void*,int,size_t*);
int sub_0ce1830(Unk_Block1047*,int,int,const void*,size_t,void*,size_t);   // r8 and the stack arg are 64-bit [V 0xce1918, 0xce1a18 div qword]
int sub_0ce1bb0(Unk_Block1047*);
int sub_0ce1df0(Unk_Block1047*,Unk_Block1047*,Unk_Params1047*,size_t*);
int sub_0ce20b0(Unk_Block1047*,Unk_Block1047*,Unk_Params1047*,size_t);
int sub_0ce3500(Unk_Block1047*,Unk_Block1047*,Unk_Params1047*);
int sub_0ce3f00(Unk_Block1047*,Unk_Block1047*,Unk_Params1047*);
