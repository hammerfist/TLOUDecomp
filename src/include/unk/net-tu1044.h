#pragma once
#include "unk/sce-net.h"
#include "unk/ndlib-io.h"
#include "../../shared/corelib/system/platform/thread-ps4.h"
#include "../../shared/corelib/system/platform/mutex-ps4.h"
#include <stdio.h>
#include <string.h>
#include <strings.h>

void sub_0c7dc10();
extern "C" unsigned long _Stoul(const char*,char**,int);
extern uint8_t g_16f77e0[];
extern const uint32_t g_11519f0[4];
int32_t sub_098cf50(void*,struct Unk_FbDataBuf*,const void*,int32_t);
void sub_09aa950(void*);
void* sub_09aa8f0(void*);
void sub_09ab000(void*,const char*);

namespace Unk_Presence {
struct State {
    bool stop,running;
    float next;
    uint32_t sequence;
    Unk_9a7fb0 socket;
    char pending[0x108];
    Unk_Mutex mutex;
};
static_assert(__builtin_offsetof(State,mutex)==0x160,"presence layout");
inline float seconds() {
    uint64_t ticks=__builtin_ia32_rdtsc()-g_1b76778;
    uint64_t hz=g_153d958;
    return float(ticks/hz)+float(ticks%hz)/float(hz);
}
inline bool separator(char c) {
    return c==' ' || c=='\n' || c=='\r';
}
inline void parseLine(char* line) {
    char* fields[256];
    int count=0;
    while (*line) {
        while (separator(*line)) ++line;
        if (!*line) break;
        fields[count++]=line;
        while (*line && !separator(*line)) ++line;
        if (*line) *line++=0;
    }
    uint8_t decoded[0x180];
    if (count==3 && !strcasecmp("presence",fields[0])) {
        if (auto* user=g_16e45e0.sub_098c170(_Stoull(fields[1],nullptr,10))) {
            int n=sub_0417200(decoded,fields[2],strlen(fields[2]));
            if (n>0) sub_098cf50(&g_16e45e0,(Unk_FbDataBuf*)user,decoded,n);
        }
    } else if (count>=3 && !strcasecmp("status",fields[0])) {
        auto* user=g_16e45e0.sub_098c170(_Stoull(fields[1],nullptr,10));
        int status=int(_Stoul(fields[2],nullptr,10));
        if (count==4 && status && sub_0417200(decoded,fields[3],strlen(fields[3]))==36 && user)
            g_16e45e0.sub_098b060(user,(const Unk_NpId*)decoded);
        if (user) user->field_10=status;
        g_16e45e0.sub_098c2d0();
    }
}
}
inline void* operator new(size_t,void* p) noexcept { return p; }
