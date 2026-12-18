// TU 1047, 0x9abd70..0x9ac68b (14 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x009abd70 sym=_ZL11sub_09abd70PcmPKcz
// @func 0x009abe30 sym=_ZL11sub_09abe30PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09abd70, sub_09abe30)

#include "unk/nd-net-block.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// @func 0x009abf50
int sub_09abf50(size_t n) {
    if (g_16fa8f8.data) {
        printf("Memory already malloc'd (%s:%d)","initMemoryBlock",17);
        return 3;
    }
    void* p=malloc(n);
    g_16fa8f8.data=p;
    if (!p) {
        g_16fa8f8.size=0;
        printf("Memory could not be malloc'd (%s:%d)","initMemoryBlock",28);
        return 3;
    }
    memset(g_16fa8f8.data,0,n);
    g_16fa8f8.size=n;
    return 0;
}

// @func 0x009abfe0
int sub_09abfe0() {
    if (g_16fa8f8.data) {
        memset(g_16fa8f8.data,0,g_16fa8f8.size);
        free(g_16fa8f8.data);
    }
    g_16fa8f8={};   // cleared even when nothing was allocated [V 0x9ac008]
    return 0;
}

// @func 0x009ac020
int sub_09ac020(void* key) {
    sub_0ce4b70(3,16,key);
    struct { uint64_t first; void* rest; } pair={*(uint64_t*)key,(char*)key+8};
    return sub_0ce4a00(3,&pair);
}
// The context is a temporary: its stack slot is reused by later locals [V 0x9ac18d/0x9ac1b5, both rsp+0x20].
struct BlockScope {
    BlockScope() { Unk_AllocContext ctx={20}; PushAllocator(&ctx,"",0,""); }
    ~BlockScope() { PopAllocator(); }
};

// @func 0x009ac070
int sub_09ac070(const void* key) {
    BlockScope scope;
    sub_0ce1720(3,0,key,16,&g_16fa908.size);
    g_16fa908.data=new char[g_16fa908.size];
    return sub_0ce1830(&g_16fa908,3,0,key,16,nullptr,0);
}

// @func 0x009ac100
int sub_09ac100() {
    BlockScope scope;
    int status=sub_0ce1bb0(&g_16fa908);
    if (g_16fa908.data) sub_0c81070(g_16fa908.data);
    return status;
}

// @func 0x009ac160
int sub_09ac160(const void* input,size_t n,void* output,size_t* written) {
    BlockScope scope;
    size_t extra;   // Q14: declared first so its slot sits above src (rsp+0x60 vs +0x50)
    Unk_Block1047 src={(void*)input,n};
    Unk_Params1047 params={6};
    extra=0;
    sub_0ce1df0(&g_16fa908,&src,&params,&extra);
    size_t size=src.size;   // Q14: read once after sub_0ce1df0, kept in rbx for both uses
    Unk_Block1047 buf;
    buf.size=extra+size;   // stored before the allocation [V 0x9ac200]
    buf.data=new char[buf.size];
    memcpy(buf.data,src.data,size);
    sub_0ce20b0(&g_16fa908,&buf,&params,size);
    int status=sub_0ce3500(&g_16fa908,&buf,&params);
    *written=buf.size;
    char* data=(char*)buf.data;   // Q14: read once for the copy and the free (rbx)
    memcpy(output,data,buf.size);
    if (data) sub_0c81070(data);
    return status;
}

// @func 0x009ac290
int sub_09ac290(const void* input,size_t n,void* output,size_t* written) {
    Unk_Params1047 params={6};   // Q14: declared before buf so buf takes the lower slot (rsp+0x10)
    Unk_Block1047 buf={(void*)input,n};
    int status=sub_0ce3f00(&g_16fa908,&buf,&params);
    *written=buf.size;
    memcpy(output,buf.data,buf.size);
    return status;
}

// @func 0x009ac310
void sub_09ac310() {
    sub_09abf50(0x5000);
    sub_0cdff70(0x10108,&g_16fa8f8);
}

// @func 0x009ac3a0
void Unk_9ac3a0::sub_09ac3a0() { sub_09ac020(data); }

// @func 0x009ac3f0
void sub_09ac3f0(void* key,const void* input,size_t n,void* output,uint32_t* written) {
    // First word of the key, then a pointer to the rest (as sub_09ac020) [V 0x9ac401/0x9ac426].
    struct { uint64_t first; void* rest; } pair;
    pair.rest=(char*)key+8;   // Q14: rest before first, the original's store order
    pair.first=*(uint64_t*)key;
    sub_09ac070(&pair);
    size_t size;
    sub_09ac160(input,n,output,&size);
    *written=size;
    sub_09ac100();
}

// @func 0x009ac500
void sub_09ac500(void* key,const void* input,size_t n,void* output,uint32_t* written) {
    // First word of the key, then a pointer to the rest (as sub_09ac020) [V 0x9ac401/0x9ac426].
    struct { uint64_t first; void* rest; } pair;
    pair.rest=(char*)key+8;   // Q14: rest before first, the original's store order
    pair.first=*(uint64_t*)key;
    sub_09ac070(&pair);
    size_t size;
    sub_09ac290(input,n,output,&size);
    *written=size;
    sub_09ac100();
}

// @func 0x009ac650
void sub_09ac650() { sub_09abfe0(); sub_0ce1130(); }
