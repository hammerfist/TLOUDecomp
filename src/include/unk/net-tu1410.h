#pragma once
#include "unk/sce-net.h"
#include "../../shared/corelib/system/platform/thread-ps4.h"
#include "../../shared/corelib/system/platform/mutex-ps4.h"
#include "unk/msg.h"
#include "unk/assert.h"
#include "unk/ndlib-io.h"
#include <stdio.h>
#include <string.h>

struct Unk_ProductConfig;
struct Unk_TextDb;
extern Unk_TextDb g_1a89460;
const char* sub_0be50f0(Unk_TextDb*,uint32_t);
Unk_ProductConfig* productConfig(void*) __asm__("_ZN14Unk_NdGameInfo11sub_09b0ec0Ev");
void* sub_0c81270(uint64_t,const Unk_AllocContext*,uint32_t);
void sub_0c81070(void*);
void sub_0c81050(void*);
void sub_0c7dc10();
void* sub_0c0c230(void*);
void sub_0c0c250(void*);
void sub_0c0c470(void*);
void* sub_0c0ca00(void*);
int sub_0c0cbd0(void*,const char*,int);

// The previous caller prototype has a zero int for the optional pointer.
// Retain the caller's symbol, but preserve full RDX on the copy path.
void insertFriend(Unk_1a92210*,const void*,const void*)
    __asm__("_ZN11Unk_1a9221011sub_0c0c5d0EPKvi");
struct Unk_1a92210Status;
void updatePresence(Unk_1a92210*,const Unk_1a92210Status*)
    __asm__("_ZN11Unk_1a9221011sub_0c0d650EPK17Unk_1a92210Status");

namespace Unk_Friends {
struct Entry {
    uint8_t dirty;
    char friendData[0xd8];
    uint8_t padD9[7];
    uint8_t data[0x60];
    int32_t status;
    uint8_t spare[0x84];
    uint64_t socialId;
    char name[128];
};
struct Recent { Unk_NpId id; int32_t status; };
struct State {
    uint32_t count,capacity;
    Entry* friends;
    uint32_t recentCount,recentCapacity;
    Recent* met;
    bool needRefresh;
    Unk_NpId id;
    uint8_t pad45[3];
    int* a;
    int* b;
    uint32_t field58,field5c;
    uint8_t data[96];
    int32_t deadline;
    bool posting;
    uint8_t padc5[11];
    Unk_Thread worker;
    bool reload;
    uint8_t padE1[15];
    Unk_Mutex lock;
    Unk_Thread metWorker;
    Unk_Mutex entryLock;
    uint8_t pad140[16];
    Unk_Thread addThread;
    uint32_t maxIds,idCount;
    Unk_NpId* ids;
    Unk_Thread fbWorker;
    uint64_t fbId;
    Unk_NpId fbUser;
    char fbName[128];
    uint32_t pad22c;
    const char* description;
    Unk_NetSession* party;
};
static_assert(sizeof(Entry)==0x250 && __builtin_offsetof(State,party)==0x238,"friend list layout");
struct NameResult { int requested; char name[128]; };

inline void resetHandle(void* p, bool mutex=false)
{
    RECON_ASSERT(((uintptr_t)p & 15)==0,"IsPointerAligned(this, kAlign16)",
                 mutex?".\\corelib/system/platform/mutex.h":".\\corelib/system/platform/thread.h",
                 mutex?"Mutex":"Thread",mutex?71:136);
    memset(p,0,mutex?32:16);
}
inline const char* title()
{
    auto* config = (uint8_t*)productConfig(g_1524a70.field_00);
    // Q14: one call per branch instead of a selected argument.
    if (config[0x1cc]&8)
        return sub_0be50f0(&g_1a89460,0x9370719d);
    return sub_0be50f0(&g_1a89460,0x99defcb5);
}
inline Entry* lookup(State* s,const char* id)
{
    for (unsigned i=0;i<s->count;i++)
        if (!strcmp(id,s->friends[i].friendData))
            return &s->friends[i];
    return nullptr;
}
inline void join(State* s)
{
    if (sub_0c82090(&s->worker)) {
        Join(&s->worker);
        Lock(&s->lock,~0u);
        memset(&s->worker,0,sizeof s->worker);   // Q14: cleared in place, without a temporary
        Unlock(&s->lock);
    }
}
}

#include <strings.h>
extern uint8_t g_16f77e0[];
int sub_09ab1b0(void*,const void*,int);
uint32_t StringToStringId(const char*,bool);

namespace Unk_Friends {
inline int now() { return *(int*)((char*)g_1524a70.field_18+0x130); }
inline void exchange(Entry& a,Entry& b)
{
    Entry t=a;
    a=b;
    b=t;
}
typedef int (*Compare)(const Entry*,const Entry*);
}
void sub_0c0d040(Unk_Friends::Entry*);
int sub_0c0d110(const Unk_Friends::Entry*,const Unk_Friends::Entry*);
Unk_Friends::Entry* sub_0c0d140(void*,const char*);
void* sub_0c0d1c0(void*);
void* sub_0c0d260(void*);
void* sub_0c0d740(void*);
void sub_0c0da90(Unk_Friends::Entry*,int,Unk_Friends::Compare,int*,unsigned);
