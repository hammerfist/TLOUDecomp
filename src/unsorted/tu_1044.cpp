// TU 1044, 0x9aa5b0..0x9ab339, 10 functions. No source path string.
// Module inferred from neighbouring ndlib/net units.
#include "unk/nd-tu-statics.h"
#include "unk/net-tu1044.h"

// @func 0x009aa5b0 sym=_ZL11sub_09aa5b0PcmPKcz
// @func 0x009aa670 sym=_ZL11sub_09aa670PKcibS0_z
ND_TU_STATIC_HELPERS(sub_09aa5b0,sub_09aa670)

using namespace Unk_Presence;

// @func 0x009aa790
void sub_09aa790(void* self)
{
    auto* p=(State*)self;
    p->stop=false;
    p->running=true;
    p->pending[0]=0;
    p->next=seconds()+3600;
    Unk_ThreadAttr attr={0x4000,0x2bb,~0u,0,"Presence Thread"};
    auto thread=CreateThread(&attr,sub_09aa8f0,p);
    sub_0c82720(&thread);
    Unk_MutexDesc desc;
    desc.field_00=0;
    sub_0c81730(&desc,nullptr);
    CreateMutex(&desc,&p->mutex);
}

// @func 0x009aa8f0
void* sub_09aa8f0(void* self)
{
    InitializeThreadAllocStack();
    sub_09aa950(self);
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x009aa920
void sub_09aa920(void* self)
{
    auto* p=(State*)self;
    p->stop=true;
    p->running=false;
    DestroyMutex(&p->mutex);
    p->socket.sub_09a82f0();
}

// @func 0x009aa950
void sub_09aa950(void* self)
{
    auto* p=(State*)self;
    auto& socket=p->socket;
    Unk_AllocContext ctx={20};
    PushAllocator(&ctx,"",0,"");
    struct Server { const char* host; int port; };
    auto* config=(uint8_t*)sub_00fad40(&g_15247e8);
    auto* servers=*(uint8_t**)(config+0xa0);
    auto* address=*(Server**)(servers+8);
    if (socket.sub_09a8460(address->host,address->port,true,true)) {
        p->running=false;
        PopAllocator();
        return;
    }
    char buffer[2048],text[256],encoded[128];
    snprintf(buffer,sizeof(buffer),"hello\n");
    socket.sub_09a8640(buffer,strlen(buffer),true);
    for (;;) {
        int ready=socket.sub_09a8340();
        if (ready<0) {
            socket.sub_09a82f0();
            p->running=false;
            PopAllocator();
            return;
        }
        if (ready) break;
        sub_0c823f0(10);
    }
    socket.sub_09a8680(buffer,sizeof(buffer),true);
    p->sequence=_Stoull(buffer,nullptr,10);
    snprintf(text,254,"name %s",g_1524a70.field_10+0x38);
    sub_09ab000(p,text);
    encoded[sub_04181f0(encoded,g_1524a70.field_10+0x38,36)]=0;
    if (g_16e45e0.m_myId) {
        snprintf(text,254,"info %lld %s 1\n",(long long)g_16e45e0.m_myId,encoded);
        socket.sub_09a8640(text,strlen(text),true);
        int n=g_16e45e0.m_numFriends;
        for (int i=0;i<n;) {
            strcpy(buffer,"friends");
            for (int j=0;j<128 && i<n;++j,++i) {
                char id[32];
                snprintf(id,sizeof(id)," %lld",(long long)g_16e45e0.sub_098b030(i)->m_id);
                strcat(buffer,id);
            }
            strcat(buffer,"\n");
            socket.sub_09a8640(buffer,strlen(buffer),true);
        }
    }
    for (;;) {
        Lock(&p->mutex,~0u);
        if (p->pending[0]) {
            int n=strlen(p->pending);
            if (socket.sub_09a8640(p->pending,n,true)==n) p->pending[0]=0;
        }
        Unlock(&p->mutex);
        int ready=socket.sub_09a8340();
        if (ready<0) break;
        if (!ready) {
            sub_0c823f0(30);
            continue;
        }
        int n=socket.sub_09a8680(buffer,sizeof(buffer),false);
        if (!n) break;
        if (n<0) {
            if (sub_0c833a0()!=35) {
                printf("err %i\n",sub_0c833a0());
                break;
            }
            sub_0c823f0(1);
            continue;
        }
        buffer[n]=0;
        char* next;
        for (auto* line=strtok_r(buffer,"\n",&next);line;line=strtok_r(nullptr,"\n",&next))
            parseLine(line);
    }
    socket.sub_09a82f0();
    p->running=false;
    if (!p->stop) {
        int n=g_16e45e0.sub_098c240();
        for (int i=0;i<n;++i)
            if (auto* user=g_16e45e0.sub_098b030(i)) user->field_10=0;
        g_16e45e0.sub_098c2d0();
    }
    PopAllocator();
}

// @func 0x009ab000
void sub_09ab000(void* self,const char* text)
{
    auto* p=(State*)self;
    uint32_t words[4];
    int len=strlen(text);
    sub_09ac940(g_11519f0,p->sequence,words);
    sub_09ace20(words,text,len);
    char line[2048];
    sprintf(line,"%s %u\n",text,words[0]+words[1]+words[2]+words[3]);
    p->socket.sub_09a8640(line,strlen(line),true);
}

// @func 0x009ab0a0
void sub_09ab0a0(void* self)
{
    if (!g_16e45e0.m_myId) return;
    auto* p=(State*)self;
    float time=seconds();
    if (time>p->next) {
        p->socket.sub_09a8640("ping\n",5,true);
        p->next=time+3600;
    }
}

// @func 0x009ab1b0
int sub_09ab1b0(void* self,const void* bytes,int size)
{
    if (!g_16e45e0.m_myId) return 0;
    auto* p=(State*)self;
    p->next=seconds()+3600;
    if (size>128) return -1;
    char encoded[176];
    encoded[sub_04181f0(encoded,bytes,size)]=0;
    Lock(&p->mutex,~0u);
    snprintf(p->pending,254,"presence %s\n",encoded);
    Unlock(&p->mutex);
    return 0;
}

// @func 0x009ab310
void sub_09ab310()
{
    auto* p=(State*)g_16f77e0;
    new (&p->socket) Unk_9a7fb0;
    memset(&p->mutex,0,sizeof(p->mutex));
}
