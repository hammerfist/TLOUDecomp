// TU 1043, 0x9a96c0..0x9aa5a6, 16 functions. No source path string.
// Module inferred from neighbouring ndlib/net units.
#include "unk/nd-tu-statics.h"
#include "unk/net-tu1043.h"

// @func 0x009a96c0 sym=_ZL11sub_09a96c0PcmPKcz
// @func 0x009a9780 sym=_ZL11sub_09a9780PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09a96c0,sub_09a9780)

using namespace Unk_SocketStats;

// @func 0x009a98e0
void sub_09a98e0(State* state)
{
    state->head=nullptr;
    state->current=0;
    memset(&state->nextUpdate,0,0x40c);
}

// @func 0x009a98a0
void sub_09a98a0(void* self)
{
    auto* state=(State*)self;
    sub_0c83080(&state->socket);
    sub_09a98e0(state);
}

// @func 0x009a9910
I32 sub_09a9910(void* self,uint16_t port)
{
    auto* state=(State*)self;
    sub_09a98e0(state);
    state->track=true;
    auto* sock=&state->socket;
    if (CreateSocket(sock,3)<0 || SetSocketOption(sock,8,1)<0 || SetSocketOption(sock,9,1)<0) {
        pulse();
        return -1;
    }
    int result=SetSocketOption(sock,0,1);
    pulse();
    return result<0?-1:bindPort(state,port);
}

// @func 0x009a9a50
I32 Unk_9a9a50::sub_09a9a50(const Unk_NetAddress* addr)
{
    auto* state=(State*)this;
    sub_09a98e0(state);
    state->track=true;
    if (CreateSocket(&state->socket,3)<0) {
        pulse();
        return -1;
    }
    int result=SetSocketOption(&state->socket,0,1);
    pulse();
    return result<0?-1:bind(state,addr);
}

// @func 0x009a9b10
I32 sub_09a9b10(void* self,uint16_t port,I32 extra)
{
    auto* state=(State*)self;
    sub_09a98e0(state);
    state->track=false;
    auto* sock=&state->socket;
    if (CreateSocket(sock,1)<0 || SetSocketOption(sock,0,1)<0 ||
        (uint8_t(extra) && SetSocketOption(sock,2,1)<0)) {
        pulse();
        return -1;
    }
    pulse();
    return bindPort(state,port);
}

// @func 0x009a9c10
I32 sub_09a9c10(void* self,const char* host,uint16_t port)
{
    auto* state=(State*)self;
    Unk_NetAddress address;
    sub_0c82fe0(&address);
    sub_09a98e0(state);
    state->track=false;
    ResolveAddressByName(&address,host,port);
    pulse();
    if (CreateSocket(&state->socket,0)<0) {
        pulse();
        return -1;
    }
    int result=sub_0c83560(&state->socket,&address);
    pulse();
    if (result>=0) return 0;
    sub_0c83620(&state->socket,2);
    sub_0c83e40(&state->socket);
    return -1;
}

// @func 0x009a9d10
int sub_09a9d10(void* self)
{
    sub_0c83e40((Unk_SocketData*)self);
    return 0;
}

// @func 0x009a9d20
bool sub_09a9d20(void* self)
{
    return now()>((State*)self)->lastReceived+0.5f;
}

// @func 0x009a9d60
void sub_09a9d60(void* self)
{
    auto* state=(State*)self;
    float time=now();
    while (state->head && time>state->head->time) {
        Pending* item=state->head;
        sub_09a9f10(self,item+1,item->size,&item->to,1);
        // Keep the link before freeing storage. Original reads it immediately after delete[].
        auto* next=item->next;
        delete[] (uint8_t*)item;
        state->head=next;
    }
    if (!(time>state->nextUpdate)) return;
    for (int d=0;d<2;++d) {
        auto* samples=state->history[d];
        for (int i=0;i<127;++i) samples[i]=samples[i+1];
        float rate=state->bytes[d]*(1.f/1024);
        if (rate>state->peak[d]) state->peak[d]=rate;
        samples[127]=rate;
        state->bytes[d]=0;
    }
    state->nextUpdate=time+1;
    state->current=1-state->current;
    for (int d=0;d<2;++d) {
        state->count[d][state->current]=0;
        state->minimum[d][state->current]=65536;
        state->maximum[d][state->current]=0;
    }
}

// @func 0x009a9f10
I32 sub_09a9f10(void* self,const void* bytes,U32 size,const Unk_NetAddress* to,U32 queued)
{
    auto* state=(State*)self;
    auto& settings=*(U32**)(g_1524a70.field_10+8);
    if (!queued && U32(rand()%100)<settings[0]) return 0;
    float delay=0;
    if (settings[1]) {
        float latency=float(settings[1]);
        delay=(0.5f*latency+sub_0c6f700()*latency)/1000;
    }
    int choice=rand();
    if (delay!=0 && !queued) {
        Unk_AllocContext ctx={20};
        auto* item=(Pending*)sub_0c812c0(sizeof(Pending)+size,&ctx,8);
        item->to.ip=to->ip;
        item->to.port=to->port;
        item->time=now()+delay;
        item->size=size;
        memcpy(item+1,bytes,size);
        Pending** link=&state->head;
        while (*link && item->time>(*link)->time) link=&(*link)->next;
        item->next=*link;
        *link=item;
        return size;
    }
    bool duplicate=U32(choice%100)<settings[2];
    I32 result=sub_0c83760(&state->socket,bytes,size,to);
    if (duplicate && !queued) sub_0c83760(&state->socket,bytes,size,to);
    if (result>0) record(state,0,result);
    return result;
}

// @func 0x009aa170
void sub_09aa170(void* self,void* context)
{
    auto* state=(State*)self;
    auto* window=(Unk_WindowContext*)context;
    sub_0ba9d50(window);
    for (int i=0;i<21;++i) {
        float y=600.f-20*i;
        sub_0ac4e40(window,0x80ffffff,100,y,484,y);
        sub_0ac4e40(window,0x80ffffff,700,y,1084,y);
    }
    for (int i=1;i<=126;++i) {
        float x=100.f+3*i;
        sub_0ac50e0(window,0xff00ff00,x,600-20*state->history[0][i],x+3,600);
        x+=600;
        sub_0ac50e0(window,0xff00ffff,x,600-20*state->history[1][i],x+3,600);
    }
    for (int d=0;d<2;++d) {
        float x=d?700:100;
        float y=600-20*state->peak[d];
        sub_0ac4e40(window,0xffff0000,x,y,x+384,y);
    }
    for (int d=0;d<2;++d) {
        int i=1-state->current;
        sub_0bada70(window,d?0xff00ffff:0xff00ff00,0,
            d?"recv: %4.2f KBps max: %4.2f KBps PPS: %i min: %i max: %i":
              "sent: %4.2f KBps max: %4.2f KBps PPS: %i min: %i max: %i",
            d?700:100,610,0.75f,0.75f,state->history[d][127],state->peak[d],
            state->count[d][i],uint16_t(state->minimum[d][i]),state->maximum[d][i]);
    }
}

// @func 0x009aa420
I32 sub_09aa420(void* self,void* bytes,U32 size,Unk_NetAddress* from)
{
    auto* state=(State*)self;
    bool track=state->track;
    int result=ReceiveFrom(&state->socket,bytes,size,from);
    if (result>0) {
        state->lastReceived=now();
        if (track) record(state,1,result);
    }
    return result;
}

// @func 0x009aa4e0
I32 sub_09aa4e0(void* self,const void* data,U32 size,bool blocking)
{
    auto* sock=(Unk_SocketData*)self;
    SetSocketOption(sock,0,!blocking);
    return sub_0c83690(sock,data,size);
}

// @func 0x009aa520
I32 sub_09aa520(void* self,void* data,U32 size,bool blocking)
{
    auto* sock=(Unk_SocketData*)self;
    SetSocketOption(sock,0,!blocking);
    I32 result=Receive(sock,data,size);
    if (result>=0 || (!blocking && sub_0c833a0()==35)) return result;
    pulse();
    sub_0c83620(sock,2);
    sub_0c83e40(sock);
    return -1;
}
