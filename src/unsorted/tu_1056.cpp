// TU 1056, 0x9b0220..0x9b0931 (9 functions), reconstructed by pending7. Path unresolved.
#include "unk/nd-tu-statics.h"
// @func 0x009b0220 sym=_ZL11sub_09b0220PcmPKcz
// @func 0x009b02e0 sym=_ZL11sub_09b02e0PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09b0220, sub_09b02e0)

#include "unk/nd-command-table.h"
#include "unk/assert.h"
#include "../shared/corelib/system/platform/thread-ps4.h"
#include "../shared/corelib/system/platform/mutex-ps4.h"
#include <string.h>
using Session=Unk_1700b30;
static Unk_Mutex* mutex(Session* p) { return (Unk_Mutex*)p->lock; }
static Unk_SocketData* client(Session* p) { return (Unk_SocketData*)p->sockets; }
static Unk_SocketData* listener(Session* p) { return (Unk_SocketData*)(p->sockets+16); }
static const char* sessionError() {
    int code=*sceNetErrnoLoc();
    if (code<=0) code=0xcf10000;
    return sub_0c86840(&code);
}

// @func 0x009b0580
void sub_09b0580(Session* p,int state) {
    if (state==2 && p->state!=2) {
        // INFERRED: one message buffer object per failure, both live for the whole block (two
        // frame slots, byte-aligned: not plain arrays, which would be 16-aligned).
        struct { char m_text[128]; } shutdownText, destroyText;
        if (int err=sub_0c83620(client(p),2)) sub_01316e0(shutdownText.m_text,"Shutdown failed (%s)",sub_0c83410(err));
        else if (int err=sub_0c83e40(client(p))) sub_01316e0(destroyText.m_text,"DestroySocket failed (%s)",sub_0c83410(err));
    }
    p->state=state;
}

// @func 0x009b0620
void sub_09b0620(Session* p) { if (p->active) p->stop=true; }

// @func 0x009b0630
void sub_09b0630(Session* p,int mode,const void* bytes,size_t size) {
    if (!p->active) return;
    Lock(mutex(p),~0u);
    if (p->state==1) {
        if (sub_0c83690(client(p),bytes,size)<0) {
            char text[128];
            sub_01316e0(text,"Send failed (%s)",sessionError());
            sub_09b0580(p,2);
        } else if (mode==1) sub_09b0580(p,2);
    }
    Unlock(mutex(p));
}

// @func 0x009b07e0
void sub_09b07e0(Session* p) {
    p->active=true;
    while (!p->stop) {
        int ready=Select(listener(p),0,1);
        sub_0c823f0(100);
        if (!ready) continue;
        Unk_NetAddress peer;
        sub_0c82fe0(&peer);
        if (int err=sub_0c83500(listener(p),client(p),&peer)) {
            char text[128];
            sub_01316e0(text,"Accept failed (%s)",sub_0c83410(err));
            break;
        }
        if (p->stop) break;
        Lock(mutex(p),~0u);
        char bytes[2049];
        bytes[0]=0;
        int n=Receive(client(p),bytes,2048);
        if (n>0) {
            p->state=1;
            bytes[n]=0;
            using Handler=void(*)(void*,char*,size_t);
            (*(Handler**)p->callback)[0](p->callback,bytes,n);
        }
        Unlock(mutex(p));
    }
    p->active=false;
    sub_0c83e40(listener(p));
    DestroyMutex(mutex(p));
    sub_0c823c0(nullptr);
}

// @func 0x009b0610
void* sub_09b0610(void* arg) { sub_09b07e0((Session*)arg); return nullptr; }

// @func 0x009b0400
void sub_09b0400(Session* p) {
    p->stop=false;
    p->state=0;
    Unk_MutexDesc desc={};
    sub_0c81730(&desc,nullptr);
    CreateMutex(&desc,mutex(p));
    CreateSocket(listener(p),0);
    Unk_NetAddress addr;
    sub_0c83010(&addr,0,p->port);
    char text[128];
    if (sub_0c83470(listener(p),&addr)) {
        sub_01316e0(text,"Bind failed (%s)",sessionError());
        return;
    }
    if (int err=sub_0c834f0(listener(p),5)) {
        sub_01316e0(text,"Listen failed (%s)",sub_0c83410(err));
        return;
    }
    Unk_ThreadAttr attr={65536,700,~0u,0};
    const char* name=p->name?p->name:"NdiThread";
    size_t n=strlen(name);
    if (n>31) n=31;
    strncpy(attr.field_14,name,n);
    attr.field_14[n]=0;
    CreateThread(&attr,sub_09b0610,p);
}
// Original function consists of a return.

// @func 0x009b0930
void sub_09b0930() {}
