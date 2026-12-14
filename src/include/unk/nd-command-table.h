#pragma once
#include "unk/ndlib-io.h"
#include "unk/sce-net.h"

struct Unk_16fa920 {
    int index, size;
    unsigned char reserved[0x4008];
    void* volatile current;
    unsigned char gap[8];
    void* data;
    unsigned char gap2[8];
    bool flag;
};
extern Unk_16fa920 g_16fa920;
void sub_09adb50(void*);
struct Unk_1700b20 { void** vtable; void* data; };
struct Unk_1700b30 {
    void** vtable;
    void* reserved;
    unsigned char lock[32];
    void* callback;
    const char* name;
    unsigned char sockets[32];
    int port;
    int state;
    volatile bool stop,active;
};
extern Unk_1700b20 g_1700b20;
extern Unk_1700b30 g_1700b30;
extern void *vt_14ea530[], *vt_14ea548[];
int sub_01316e0(char*,const char*,...);
