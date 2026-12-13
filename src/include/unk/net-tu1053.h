#pragma once
#include "unk/sce-net.h"
#include "unk/assert.h"
#include <stdio.h>
#include <string.h>
#define MAIL_PATH "c:/perforce/discbot02/t1ps4final-1.11/shared/src/ndlib/netbridge/mail.cpp"

extern const char* g_15248e0;
extern int32_t g_15248e8;
extern uint32_t (*g_1700570)(char*,uint32_t,bool);
extern Unk_SocketData g_1700578;
extern volatile uint64_t g_1700590;
extern uint64_t g_17005a0;
extern uint8_t g_17005b0;
extern uint32_t g_17005b4;
extern char g_17005c0[5][64];
extern const char g_1153221[],
                  g_1153281[],
                  g_11532e2[],
                  g_115331c[],
                  g_1153356[],
                  g_1153383[],
                  g_11533b7[],
                  g_11533ef[],
                  g_1153421[],
                  g_1153440[],
                  g_11534c8[],
                  g_115351b[],
                  g_1153551[],
                  g_1153583[],
                  g_11535b8[],
                  g_1153615[],
                  g_115329a[],
                  g_115345b[],
                  g_1153630[],
                  g_1152d64[],
                  g_11532b8[];
int sub_09ae880(char*,int,const char*,int,uint32_t*);
void sub_09af280();

namespace Unk_Mail {
inline const char* user() {
    return *(const char**)((uint8_t*)g_1524a70.field_00+0x2f58);
}
inline bool active() { return (g_17005b0&1)!=0; }
inline void transmit(const char* text) {
    sub_0c83690(&g_1700578,text,strlen(text));
}
inline int receive(char* text) {
    int n=Receive(&g_1700578,text,4096);
    text[n]=0;
    return n;
}
inline void exchange(const char* sent,char* response,const char* expected,const char* step) {
    transmit(sent);
    receive(response);
    if (strncmp(response,expected,4))
        printf("<MAIL> Error sending %s message.\nSEND={%s}\nRECV={%s}\n",step,sent,response);
}
inline int encode(char* out,const uint8_t* src,int length) {
    const char* map="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    int n=0;
    for (int i=0;i<length;i+=3) {
        int left=length-i;
        if (left<3)
            RECON_ASSERT(n+4<4096,"numBytesInOutputBuf + 4 < outputBufSize",MAIL_PATH,"base64_encode",left==1?0x69:0x79);
        uint32_t word=src[i]<<16;
        if (left>=2) word|=src[i+1]<<8;
        if (left>=3) word|=src[i+2];
        out[n++]=map[word>>18];
        out[n++]=map[(word>>12)&63];
        out[n++]=left>=2?map[(word>>6)&63]:'=';
        out[n++]=left>=3?map[word&63]:'=';
    }
    out[n++]='\n';
    return n;
}
inline void report(const char* recipient,const char* title,const char* message) {
    sub_09ade50(recipient,title,0,0);
    sub_09ae6e0(message,strlen(message),0);
    sub_09af050();
}
}
