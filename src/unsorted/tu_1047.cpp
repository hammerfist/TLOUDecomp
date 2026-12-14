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
    g_16fa8f8.data=malloc(n);
    if (!g_16fa8f8.data) {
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
        g_16fa8f8={};
    }
    return 0;
}

// @func 0x009ac020
int sub_09ac020(void* key) {
    sub_0ce4b70(3,16,key);
    struct { uint64_t first; void* rest; } pair={*(uint64_t*)key,(char*)key+8};
    return sub_0ce4a00(3,&pair);
}
struct BlockScope {
    Unk_AllocContext ctx;
    BlockScope():ctx{20} { PushAllocator(&ctx,"",0,""); }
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
    Unk_Block1047 src={(void*)input,n};
    Unk_Params1047 params={6};
    size_t extra=0;
    sub_0ce1df0(&g_16fa908,&src,&params,&extra);
    Unk_Block1047 buf={new char[src.size+extra],src.size+extra};
    memcpy(buf.data,src.data,src.size);
    sub_0ce20b0(&g_16fa908,&buf,&params,src.size);
    int status=sub_0ce3500(&g_16fa908,&buf,&params);
    *written=buf.size;
    memcpy(output,buf.data,buf.size);
    if (buf.data) sub_0c81070(buf.data);
    return status;
}

// @func 0x009ac290
int sub_09ac290(const void* input,size_t n,void* output,size_t* written) {
    Unk_Block1047 buf={(void*)input,n};
    Unk_Params1047 params={6};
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
    uint8_t copy[16];
    memcpy(copy,key,sizeof copy);
    sub_09ac070(copy);
    size_t size;
    sub_09ac160(input,n,output,&size);
    *written=size;
    sub_09ac100();
}

// @func 0x009ac500
void sub_09ac500(void* key,const void* input,size_t n,void* output,uint32_t* written) {
    uint8_t copy[16];
    memcpy(copy,key,sizeof copy);
    sub_09ac070(copy);
    size_t size;
    sub_09ac290(input,n,output,&size);
    *written=size;
    sub_09ac100();
}

// @func 0x009ac650
void sub_09ac650() { sub_09abfe0(); sub_0ce1130(); }
