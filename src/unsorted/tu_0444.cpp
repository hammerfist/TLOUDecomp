// TU 444 (game/net), no source path. Reconstructed by netlead.
#include "unk/net-unit-444.h"

using namespace Unk_Leaderboard;

// @func 0x00416390
void sub_0416390(void* p)
{
    Board& b=*(Board*)p;
    initThread(&b.pageThread);
    initThread(&b.compareThread);
    for (auto& job:b.jobs) initThread(&job.thread);
    clear(b);
}

// @func 0x004165e0
I32 sub_04165e0(void* p)
{
    Board& b=*(Board*)p;
    memcpy(&b.self,g_15dee08+0x38,36);
    b.total=0;
    b.pageRows=alloc<Row>(10);
    b.pageStats=alloc<Stats>(10);
    b.names=alloc<Name>(101);
    b.results=alloc<Row>(101);
    b.stats=alloc<Stats>(101);
    clear(b);
    b.refresh=false;
    b.ready=true;
    b.field50=0;
    return 0;
}

// @func 0x00416760
I32 sub_0416760(void* p,U32 key,U64 score,const U32* stats)
{
    Board& b=*(Board*)p;
    for (uintptr_t i=0;i<4;++i) {
        Job& job=b.jobs[i];
        if (sub_0c82090(&job.thread)) continue;
        memcpy(&job.stats,stats,64);
        job.score=score;
        job.key=key;
        Unk_ThreadAttr attr={0x8000,0x2bb,~0u,0,"Score"};
        job.thread=CreateThread(&attr,sub_0416880,(void*)i);
        return 0;
    }
    return -1;
}

// @func 0x00416880
void* sub_0416880(void* index)
{
    InitializeThreadAllocStack();
    Board& b=global();
    Job& job=b.jobs[(uintptr_t)index];
    Unk_9a7fb0 socket;
    if (!connectBoard(socket)) {
        char encoded[96],line[256];
        int n=64;
        while (n>1 && !((U8*)&job.stats)[n-1]) --n;
        sub_04181f0(encoded,&job.stats,n);
        snprintf(line,254,"leaderboard-update %i %s %lld %s\n",job.key,b.self.text,
                 (long long)job.score,encoded);
        socket.sub_09a8f60(line,strlen(line));
        socket.sub_09a8fb0(line);
        socket.sub_09a82f0();
    }
    job.thread={};
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x004169e0
I32 sub_04169e0(void* p)
{
    Board& b=*(Board*)p;
    release(b.pageRows);
    release(b.pageStats);
    release(b.names);
    release(b.results);
    release(b.stats);
    return 0;
}

// @func 0x00416b30
I32 sub_0416b30(void*) { return 0; }

// @func 0x00416b40
bool sub_0416b40(void* p)
{
    Board& b=*(Board*)p;
    return sub_0c82090(&b.pageThread) || sub_0c82090(&b.compareThread);
}

// @func 0x00416b70
bool sub_0416b70(void* p,U32 key,int page)
{
    Board& b=*(Board*)p;
    if (!sub_0416b40(p)) {
        b.key=key;
        b.requested=page;
        Unk_ThreadAttr attr={0x8000,0x2bb,~0u,0,"Page"};
        b.pageThread=CreateThread(&attr,sub_0416bf0,nullptr);
    }
    return false;
}

// @func 0x00416bf0
void* sub_0416bf0(void*)
{
    InitializeThreadAllocStack();
    sub_0417340(&global());
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x00416c20
I32 sub_0416c20(void* p,I32 key)
{
    Board& b=*(Board*)p;
    if (!sub_0416b40(p)) {
        b.compareKey=key;
        Unk_ThreadAttr attr={0x8000,0x2bb,~0u,0,"Compare"};
        b.compareThread=CreateThread(&attr,sub_0416cc0,nullptr);
    }
    return 0;
}

// @func 0x00416cc0
void* sub_0416cc0(void*)
{
    InitializeThreadAllocStack();
    sub_0417b20(&global());
    sub_0c7dc10();
    sub_0c823c0(nullptr);
    return nullptr;
}

// @func 0x00416cf0
int sub_0416cf0(void* p) { return (((Board*)p)->total-1)/10; }

// @func 0x00416d10
int sub_0416d10(void*,U32 key,U32 count,const Name* names,Row* rows,Stats* stats)
{
    Unk_9a7fb0 socket;
    if (connectBoard(socket)) return -1;
    I32 results=0;
    for (U32 i=0;i<count;) {
        char command[512],reply[2049];
        snprintf(command,256,"leaderboard-get %i 1",key);
        for (int j=0;j<16 && i<count;++j,++i) {
            strcat(command," ");
            strcat(command,names[i].text);
        }
        strcat(command,"\n");
        socket.sub_09a8f60(command,strlen(command));
        I32 carry=0;
        bool more=true;
        while (more) {
            int n=socket.sub_09a8fb0(reply+carry);
            if (n<=0) { results=-1; break; }
            int available=n+carry;
            reply[available]=0;
            while (available>0) {
                int end=0;
                while (end<available && reply[end] && reply[end]!='\n') ++end;
                if (!reply[end] || !end) { more=false; break; }
                if (reply[end]!='\n') { carry+=n; break; }
                reply[end]=0;
                if (reply[0]=='+') {
                    char* state;
                    char* rank=strtok_r(reply+1," ",&state);
                    char* name=strtok_r(nullptr," ",&state);
                    char* score=strtok_r(nullptr," ",&state);
                    char* payload=strtok_r(nullptr," ",&state);
                    if (rank && name && score && payload) {
                        Row& r=rows[results];
                        strcpy(r.name,name);
                        r.rank=_Stoull(rank,nullptr,10)+1;
                        r.score=_Stoull(score,nullptr,10);
                        // Four 32-byte stores at 0x41707x despite the 64-byte stride.
                        memset(stats+results,0,128);
                        sub_0417200(stats+results,payload,strlen(payload));
                        ++results;
                    }
                }
                available-=end+1;
                memmove(reply,reply+end+1,available);
                // The image subtracts each consumed line from both counters.
                carry-=end+1;
            }
        }
    }
    socket.sub_09a82f0();
    return results;
}

// @func 0x00417200
int sub_0417200(void* dest,const char* src,size_t size)
{
    auto* out=(U8*)dest;
    unsigned phase=0;
    if (!size) size=0xffffffffu;
    while (size-- && *src && *src!='=') {
        U8 c=*src++;
        if (c=='\n' || c=='\r') continue;
        // ASCII lookup table at 0x119dcd0 includes two alternate characters.
        int v=c>='A' && c<='Z' ? c-'A' :
              c>='a' && c<='z' ? c-'a'+26 :
              c>='0' && c<='9' ? c-'0'+52 :
              c=='+' || c=='*' ? 62 : c=='/' || c=='-' ? 63 : -1;
        switch (phase) {
        case 0: *out=U32(v)<<2; break;
        case 1: *out++|=U32(v)>>4; *out=U32(v)<<4; break;
        case 2: *out++|=U32(v)>>2; *out=U32(v)<<6; break;
        case 3: *out++|=v; break;
        }
        phase=(phase+1)&3;
    }
    return out-(U8*)dest;
}

// @func 0x00417340
int sub_0417340(void* p)
{
    Board& b=*(Board*)p;
    I32 page=b.requested;
    b.total=b.shown=0;
    if (b.friends) {
        U32 count=collect(b);
        b.total=sub_0416d10(p,b.key,count,b.names,b.results,b.stats);
        if (!b.total || b.total==~0u) b.shown=0;
        else {
            bool changed;
            do {
                changed=false;
                for (U32 i=1;i<b.total;++i) {
                    if (b.results[i-1].rank<=b.results[i].rank) continue;
                    Row row=b.results[i-1];
                    b.results[i-1]=b.results[i];
                    b.results[i]=row;
                    Stats data=b.stats[i-1];
                    b.stats[i-1]=b.stats[i];
                    b.stats[i]=data;
                    changed=true;
                }
            } while (changed);
            U32 mine=0;
            for (U32 i=0;i<b.total;++i)
                if (!strcmp(b.results[i].name,b.self.text)) mine=i;
            int last=(b.total-1)/10;
            b.page=page==-1 ? int(mine/10) : page>last ? last : page;
            b.shown=0;
            for (U32 i=0;i<b.total;++i) {
                if (i<U32(b.page)*10 || b.shown>=10) continue;
                b.pageRows[b.shown]=b.results[i];
                b.pageStats[b.shown]=b.stats[i];
                ++b.shown;
            }
        }
    } else {
        if (page==-1) {
            b.names[0]=b.self;
            int n=sub_0416d10(p,b.key,1,b.names,b.results,b.stats);
            page=n>0 ? (b.results[0].rank-1)/10 : 0;
        }
        b.page=page;
        range(b,b.key,U32(page)*10,U32(page)*10+9,false);
    }
    b.pageThread={};
    return 0;
}

// @func 0x00417b20
int sub_0417b20(void* p)
{
    Board& b=*(Board*)p;
    b.total=b.shown=0;
    U32 n=collect(b);
    b.total=sub_0416d10(p,b.compareKey,n,b.names,b.results,b.stats);
    if (b.total==~0u) sub_0418730(g_15dee08,true);
    else if (!b.total) b.shown=0;
    else {
        float sum=0;
        for (U32 i=0;i<b.total;++i) {
            if (!strcmp(b.results[i].name,b.self.text)) b.rank=b.results[i].rank;
            sum+=float((I64)b.results[i].score);
        }
        b.mean=b.meanCopy=sum/float(b.total);
    }
    range(b,b.compareKey,0,1,true);
    b.count=b.total;
    b.compareThread={};
    return 0;
}

// @func 0x00417fb0
int sub_0417fb0(void* p) { return ((Board*)p)->shown; }

// @func 0x00417fc0
const char* sub_0417fc0(void* p,int index)
{
    Board& b=*(Board*)p;
    return index<b.shown ? b.pageRows[index].name : nullptr;
}

// @func 0x00417fe0
const U32* sub_0417fe0(void* p,int index)
{
    Board& b=*(Board*)p;
    return index<b.shown ? b.pageStats[index].words : nullptr;
}

// @func 0x00418000
I32 sub_0418000(void*,const char*) { return 0; }

// @func 0x00418010
bool sub_0418010(void*) { return true; }

// @func 0x00418020
bool sub_0418020(void* p) { return ((Board*)p)->field50!=0; }

// @func 0x00418030
bool sub_0418030(void* p) { return ((Board*)p)->field54; }

// @func 0x00418040
void sub_0418040(void*)
{
    Board& b=global();
    if (!sub_0416b40(&b)) {
        if (b.selection>0) b.selection--;
        else b.selection=3;
    }
}

// @func 0x004180a0
void sub_04180a0(void*)
{
    Board& b=global();
    if (!sub_0416b40(&b)) {
        if (b.selection<3) b.selection++;
        else b.selection=0;
    }
}

// @func 0x00418100
void sub_0418100(void*)
{
    Board& b=global();
    if (!sub_0416b40(&b)) b.friends=!b.friends;
}

// @func 0x00418140
void sub_0418140(void*)
{
    Board& b=global();
    if (!sub_0416b40(&b)) b.refresh=true;
}

// @func 0x00418180
void sub_0418180()
{
    sub_0317ea0(g_158d680,0xd1683525,sub_0418040,0);
    sub_0317ea0(g_158d680,0x035e68ef,sub_04180a0,0);
    sub_0317ea0(g_158d680,0xcacfc66d,sub_0418100,0);
    sub_0317ea0(g_158d680,0x61f5718d,sub_0418140,0);
}

// @func 0x004181f0
int sub_04181f0(char* dst,const void* source,size_t size)
{
    static const char table[]="ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    const U8* src=(const U8*)source;
    char* out=dst;
    while (size>=3) {
        *out++=table[src[0]>>2];
        *out++=table[((src[0]&3)<<4)|(src[1]>>4)];
        *out++=table[((src[1]&15)<<2)|(src[2]>>6)];
        *out++=table[src[2]&63];
        size-=3;
        src+=3;
    }
    if (size) {
        *out++=table[src[0]>>2];
        *out++=table[((src[0]&3)<<4)|(size==2 ? src[1]>>4 : 0)];
        *out++=size==2 ? table[(src[1]&15)<<2] : '=';
        *out++='=';
    }
    *out=0;
    return out-dst;
}

// @func 0x004182d0
void sub_04182d0()
{
    g_15deba4=0;
    sub_0416390(&global());
}
