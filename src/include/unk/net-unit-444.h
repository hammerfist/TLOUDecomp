#pragma once
// TU 444 inferred field layouts and declarations.
#include "unk/sce-net.h"
#include "unk/ndlib-io.h"
#include "unk/corelib-memory.h"
#include "unk/startup.h"
#include "../../shared/corelib/system/platform/thread-ps4.h"
#include <stdio.h>
#include <string.h>

extern U8 g_15debb0[], g_15dee08[], g_158d680[];
extern U32 g_15deba4;
void sub_0c7dc10();
void sub_0317ea0(void*,U32,void(*)(void*),U32);
void sub_0418730(void*,bool);
void* sub_0416880(void*);
void* sub_0416bf0(void*);
void* sub_0416cc0(void*);
int sub_0417340(void*);
int sub_0417b20(void*);

namespace Unk_Leaderboard {
struct Name { char text[36]; };
struct Row {
    char name[0x5c];
    U32 rank;
    U8 pad[16];
    U64 score;
    U8 tail[8];
};
struct Stats { U32 words[16]; };
struct Job {
    Unk_Thread thread;
    U32 key, pad;
    U64 score;
    Stats stats;
};
struct Board {
    Name self;
    U32 total;
    Row* pageRows;
    Stats* pageStats;
    Name* names;
    Row* results;
    Stats* stats;
    U32 field50;
    bool field54;
    Unk_Thread pageThread;
    U32 key;
    I32 requested;
    U8 reserved[8];
    Unk_Thread compareThread;
    U32 compareKey;
    U8 pad94[12];
    I32 shown, page;
    float mean, meanCopy;
    U32 rank, count, value;
    bool ready;
    I32 selection;
    bool friends, refresh;
    Job jobs[4];
};
static_assert(sizeof(Row)==128 && __builtin_offsetof(Board,jobs)==0xd0 &&
              sizeof(Board)==0x250,"leaderboard offsets");
inline Board& global() { return *(Board*)g_15debb0; }
inline void initThread(Unk_Thread* t) {
    RECON_ASSERT(((uintptr_t)t&15)==0,"IsPointerAligned(this, kAlign16)",
                 "../../shared/src\\corelib/system/platform/thread.h","Thread",0x88);
    *t={};
}
inline void clear(Board& b) {
    b.total=0;
    b.selection=0;
    memset(b.jobs,0,sizeof(b.jobs));
    b.friends=false;
    memset(&b.pageThread,0,32);
    b.shown=0;
    b.page=-1;
}
template<class T> inline T* alloc(unsigned count) {
    Unk_AllocContext c={0x14};
    return (T*)::operator new[](count*sizeof(T),&c,16);
}
template<class T> inline void release(T*& p) {
    if (p) {
        sub_0c7cfe0("",0,"");
        Unk_AllocContext c={0x14};
        sub_0c7e290(&c);
        if (p) ::operator delete[](p);
        p=nullptr;
    }
}
inline int connectBoard(Unk_9a7fb0& socket) {
    U8* config=(U8*)sub_00fad40(&g_15247e8);
    U8* list=*(U8**)(config+0x98);
    U8* entry=*(U8**)(list+8);
    return socket.sub_09a8900(*(const char**)entry,*(U16*)(entry+8),"leaderboard-server");
}
inline U32 collect(Board& b) {
    auto* data=(U8*)&g_1a92210;
    auto* thread=(Unk_Thread*)(data+0xd0);
    U32 count=0;
    while (!sub_0c82090(thread) && count<*(U32*)data && count<=100) {
        auto* names=b.names;
        U8* item=sub_0c82090(thread) || count>=*(U32*)data ?
                 nullptr : *(U8**)(data+8)+count*0x250;
        memcpy(names+count,item+1,36);
        ++count;
    }
    b.names[count++]=b.self;
    return count;
}
inline void range(Board& b,U32 key,U32 first,U32 last,bool compare) {
    Unk_9a7fb0 socket;
    if (connectBoard(socket)) return;
    char command[256], reply[2048];
    snprintf(command,256,"leaderboard-range %i %i %i 1\n",key,first,last);
    socket.sub_09a8f60(command,strlen(command));
    b.shown=0;
    int carry=0;
    for (;;) {
        int n=socket.sub_09a8fb0(reply+carry);
        if (n<=0) break;
        int available=carry+n;
        while (available>0) {
            int end=0;
            while (end<available && reply[end] && reply[end]!='\n') ++end;
            if (end==available) { carry+=n; break; }
            reply[end]=0;
            if (reply[0]=='+') {
                char* state;
                char* name=strtok_r(reply+1," ",&state);
                char* score=strtok_r(nullptr," ",&state);
                char* payload=strtok_r(nullptr," ",&state);
                if (name && !score && !payload) b.total=_Stoull(name,nullptr,10);
                if (name && score && payload) {
                    if (compare) b.value=_Stoull(score,nullptr,10);
                    else {
                        Row& r=b.pageRows[b.shown];
                        strcpy(r.name,name);
                        r.rank=first+1+b.shown;
                        r.score=_Stoull(score,nullptr,10);
                        Stats* stats=b.pageStats+b.shown;
                        memset(stats,0,sizeof(Stats));
                        sub_0417200(stats,payload,strlen(payload));
                    }
                    ++b.shown;
                }
            }
            available-=end+1;
            memmove(reply,reply+end+1,available);
            carry=0;
        }
        if (!available) break;
    }
    socket.sub_09a82f0();
}
}
