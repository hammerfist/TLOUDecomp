#pragma once
#include "unk/sce-net.h"
#include "unk/ndlib-io.h"
#include "unk/startup.h"

extern U8 g_1a926a8[];
bool sub_0c0e4e0(void*,void*,bool);
bool sub_0c0e3c0(void*,bool);
bool sub_09b32f0();
extern struct Unk_GameData g_1647420;
char* sub_0809680(Unk_GameData*);
const char* sub_0997a20();
void* sub_0991aa0(const char*,const char*,const char*,char*,void*);
Unk_ProductConfig* productConfig(void*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");
// sub_0995ef0 tests EAX returned from the final sub_0c09520 call.
// The shared declaration of this member has a void return.
int queryCommerce(Unk_WebApi*,const char*,I32,const char*const*)
    __asm__("_ZN10Unk_WebApi11sub_0c0ab00EPKciPKS1_");
int sub_0995990(void*);   // returns 0 (xor eax,eax)
namespace Unk_Catalog {
struct Item {
    char *label,*name,*image,*extra,*price;
    bool flag;
    U8 pad[7];
};
struct State {
    bool idle,pending,ready;
    U8 pad[5];
    Item items[256];
    I32 count,mode;
    char prices[3][0x400];
    bool hasPrice;
};
static_assert(sizeof(Item)==0x30 && __builtin_offsetof(State,hasPrice)==0x3c10,"catalog layout");
inline void begin() {
    Unk_AllocContext ctx={20};
    PushAllocator(&ctx,"",0,"");
}
inline int query(const char** ids,I32 n) {
    char service[16];
    sprintf(service,"%d",*(I32*)((U8*)productConfig(g_1524a70.field_00)+12));
    return queryCommerce(&g_1a92110,service,n,ids);
}
}
