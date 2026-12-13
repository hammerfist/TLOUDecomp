#pragma once
#include "unk/sce-net.h"
#include "unk/msg.h"
#include <stdlib.h>
#include <string.h>

struct Unk_WindowContext;
void sub_0ba9d50(Unk_WindowContext*);
void sub_0ac4e40(Unk_WindowContext*,uint32_t,float,float,float,float);
void sub_0ac50e0(Unk_WindowContext*,uint32_t,float,float,float,float);
void sub_0bada70(Unk_WindowContext*,uint32_t,uint32_t,const char*,float,float,float,float,...);
float sub_0c6f700();
int32_t sub_09a9f10(void*,const void*,uint32_t,const Unk_NetAddress*,uint32_t);

namespace Unk_SocketStats {
using I32=int32_t;
using U32=uint32_t;
struct Pending {
    Unk_NetAddress to;
    float time;
    U32 size;
    Pending* next;
};
struct State {
    Unk_SocketData socket;
    U32 unknown;
    bool track;
    I32 total[2];
    I32 current;
    I32 count[2][2],minimum[2][2],maximum[2][2];
    I32 bytes[2];
    float nextUpdate,peak[2],history[2][128];
    float lastReceived;
    Pending* head;
};
static_assert(sizeof(Pending)==32 && __builtin_offsetof(State,head)==0x468,"queue layout");
inline void pulse() {
    sub_0c84ff0(22,1);
    sub_0c84ff0(22,0);
}
inline float now() {
    return *(I32*)((uint8_t*)g_1524a70.field_18+0x130)/300.f;
}
inline void record(State* state,I32 direction,I32 bytes) {
    I32 size=bytes+52;
    I32 slot=state->current;
    ++state->count[direction][slot];
    state->total[direction]+=size;
    state->bytes[direction]+=size;
    if (size<state->minimum[direction][slot]) state->minimum[direction][slot]=size;
    if (size>state->maximum[direction][slot]) state->maximum[direction][slot]=size;
}
inline int bind(State* state,const Unk_NetAddress* addr) {
    if (sub_0c83470(&state->socket,addr)>=0) return 0;
    pulse();
    return -1;
}
inline int bindPort(State* state,uint16_t port) {
    Unk_NetAddress address;
    sub_0c83010(&address,g_119bf98,port);
    return bind(state,&address);
}
}
